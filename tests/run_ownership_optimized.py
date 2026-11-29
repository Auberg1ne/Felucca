#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the frozen functional reference, optimized representation and staged
candidate. Outputs only to a new external directory. Never commits or builds FM1."""
import argparse,concurrent.futures,json,pathlib,subprocess
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--reference-tree',required=True,type=pathlib.Path);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[1];o=a.out.resolve();b=a.reference_tree.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
base='1ac20c8216f8d8f43166973e38e6b586bb933204'
for file in ['ownership_shadow.h','seq.c','midi_control.c','input_observer.h','voice_lifecycle.h','fx.c','voice.c']:
 name='firmware/src/'+file;assert (b/name).read_bytes()==subprocess.check_output(['git','show',base+':'+name],cwd=r),name
f=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all']
legacy=['-fno-sanitize=signed-integer-overflow,shift'];on=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1'];stage=on+['-DFELUCCA_STAGED_INPUT=1']
settings={'reference':on+[f'-DSHADOW_UI_SOURCE="{b}/tests/ui_test.c"'],'off':[],'optimized':on,'staged':stage,'all':stage+['-DFELUCCA_INPUT_OBSERVER=1','-DFELUCCA_VOICE_OBSERVER=1']}
def build(n,src,flags):
 cmd=f+flags+[src,'-lm','-o',str(o/n)];(o/(n+'.command.json')).write_text(json.dumps(cmd))
 with (o/(n+'-build.log')).open('w') as log:subprocess.run(cmd,cwd=r,stdout=log,stderr=subprocess.STDOUT,check=True)
 return o/n
def run(exe,args=()):return subprocess.run([str(exe),*map(str,args)],cwd=r,capture_output=True,check=True)
for n,src in [('metadata','tests/ownership_shadow_metadata_test.c'),('indices','tests/ownership_index_test.c')]:
 exe=build(n,src,[]);z=run(exe);zz=run(exe);assert(z.stdout,z.stderr)==(zz.stdout,zz.stderr);(o/(n+'.log')).write_bytes(z.stdout+z.stderr)
exe=build('pure','tests/staged_input_test.c',stage);z=run(exe,['pure']);(o/'pure.log').write_bytes(z.stdout+z.stderr)
def cases(item):
 name,flags=item;results={}
 for label,src in [('actual','ownership_shadow_test.c'),('pending','ownership_shadow_pending_test.c'),('overlap','ownership_shadow_overlap_test.c')]:
  exe=build(name+'-'+label,'tests/'+src,flags+legacy);z=run(exe);(o/(name+'-'+label+'.log')).write_bytes(z.stdout+z.stderr);results[label]=[v.decode() for v in z.stdout.splitlines() if v.startswith(b'PCM/state=')]
 if name!='off':
  exe=build(name+'-eq','tests/ownership_equivalence_test.c',flags+legacy);z=run(exe);zz=run(exe);assert(z.stdout,z.stderr)==(zz.stdout,zz.stderr);(o/(name+'-eq.log')).write_bytes(z.stdout+z.stderr);results['projection']=[v.decode() for v in z.stdout.splitlines() if v.startswith(b'EQ ')]
  exe=build(name+'-admission','tests/staged_input_test.c',flags+legacy);z=run(exe);(o/(name+'-admission.log')).write_bytes(z.stdout+z.stderr);results['admission']=z.stdout.decode().strip()
 return name,results
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:res=dict(pool.map(cases,settings.items()))
for key in ['actual','pending','overlap']:
 assert len({tuple(v[key]) for v in res.values()})==1,key
assert len({tuple(v['projection']) for k,v in res.items() if k!='off'})==1
assert len({v['admission'] for k,v in res.items() if k!='off'})==1
cpus={n:build('cpu-'+n,'tests/ownership_shadow_cpu2_test.c',flags+legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread']) for n,flags in [('reference',settings['reference']),('optimized',on),('staged',stage)]}
# CPU2 test uses hostsim.c rather than UI, so the reference is compiled by its
# archived source explicitly through a generated copy with an absolute include.
s=(r/'tests/ownership_shadow_cpu2_test.c').read_text().replace('#include "hostsim.c"',f'#include "{b}/tests/hostsim.c"');(o/'cpu-reference.c').write_text(s)
cpus['reference']=build('cpu-reference-real',str(o/'cpu-reference.c'),on+legacy+['-DFELUCCA_GRAIN_ONLY=0','-pthread'])
count=0
for failure in range(4):
 for mask in ['1','3','5','10','12','rot','auto']:
  zz=[run(exe,[failure,mask]) for exe in cpus.values()];assert len({z.stdout for z in zz})==1,(failure,mask);(o/f'cpu-{failure}-{mask}.log').write_bytes(zz[-1].stdout+zz[-1].stderr);count+=1
summary={'metadata':'strict/repeated PASS','indices':'strict/repeated PASS','pure_stage':'strict PASS','pcm':{n:{k:v for k,v in d.items() if k!='projection'} for n,d in res.items()},'projection_snapshots':len(res['reference']['projection']),'cpu2_triplets':count}
(o/'results.json').write_text(json.dumps(summary,indent=2)+'\n');print((o/'results.json').read_text())
