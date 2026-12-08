#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exact P5.0 parent MEMORY compatibility and native sections, no target claims."""
import argparse,pathlib,subprocess,json,hashlib,os,re
p=argparse.ArgumentParser();p.add_argument('--parent-tree',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[1];b=a.parent_tree.resolve();o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(cmd,name,cwd=r,env=None):
 q=subprocess.run(list(map(str,cmd)),cwd=cwd,env=env,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert not q.returncode,(name,q.stderr[-3000:]);return q.stdout
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='13da3e5e3be454c25f1981eb1ded90386bcefe64'
assert not subprocess.check_output(['git','status','--porcelain'],cwd=b,text=True).strip()
owned=['-DFELUCCA_VOICE_LIFECYCLE=1','-DFELUCCA_OWNERSHIP_SHADOW=1','-DFELUCCA_STAGED_INPUT=1','-DFELUCCA_OWNED_INPUT_TEST=1','-DFELUCCA_OWNED_RELEASE_TEST=1','-DFELUCCA_OWNERSHIP_LIFECYCLE_TEST=1']
on=['-DFELUCCA_GRAINSTORM_SEQUENCE=1','-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1',*owned]
common=['cc','-O1','-g','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests','-fsanitize=address,undefined','-fno-sanitize-recover=all'];legacy=['-fno-sanitize=signed-integer-overflow,shift'];res={}
s=(r/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(r/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s)
# Exact parent plus enabled-but-idle A1: all96 C0/25/50/100 PCM/RNG/grain/decoder
# histories and four-track cases must match, even though hooks are compiled in.
for name,tree,flags in [('parent',b,[x for x in on if not x.startswith('-DFELUCCA_GRAINSTORM_SEQUENCE')]),('on',r,on)]:
 run(common+legacy+flags+['-DGRANULAR_QUALITY_LEGACY_SHORT_PROBE=1','-DGRANULAR_QUALITY_UI_SOURCE="'+str(tree/'tests/ui_test.c')+'"','tests/granular_quality_test.c','-lm','-o',o/('pcm-'+name)],'pcm-build-'+name)
res['pcm_pairs']={}
for amount in [0,25,50,100]:
 for kind in range(4):
  for case in range(6):
   pair=[]
   for name in ['parent','on']:
    path=o/(name+'.pcm');out=run([o/('pcm-'+name),str(kind),str(case),path],f'pcm-{name}-{amount}-{kind}-{case}',env={**os.environ,'GRC_VALUE':str(amount)});pair.append((out,sha(path)))
   assert pair[0]==pair[1];res['pcm_pairs'][f'{amount}/{kind}/{case}']={'record':json.loads(pair[0][0]),'sha256':pair[0][1]}
# Complete production TU native compiler assembly, including all data definitions.
for owned_mode in [0,1,2]:
 outputs=[]
 for name,tree in [('parent',b),('off',r)]:
  dest=o/f'{name}-{owned_mode}.s';run(['cc','-Os','-S','-w','-Wno-implicit-function-declaration','-fno-ident','-DFELUCCA_SLICE=0','-DFELUCCA_ICONS=0','-Ifirmware/hal','-Ifirmware/src','-Ibuild/gen',*(["-DFELUCCA_GRAINSTORM_ALPHA=1","-DFELUCCA_GRAINSTORM_HOLD=1","-DFELUCCA_GRAINSTORM_RELEASE=1","-DFELUCCA_GRAINSTORM_COUNTERPOINT=1","-DFELUCCA_GRAINSTORM_CONDUCTOR=1","-DFELUCCA_GRAINSTORM_MOTION=1","-DFELUCCA_GRAINSTORM_CHAOS=1","-DFELUCCA_GRAINSTORM_SPACE=1","-DFELUCCA_GRAINSTORM_CONDUCTING=1","-DFELUCCA_GRAINSTORM_MEMORY=1","-DFELUCCA_GRAINSTORM_MORPH=1",*owned] if owned_mode else []),*(["-DFELUCCA_TARGET_T2=1","-DFELUCCA_TARGET_T3=1"] if owned_mode==2 else []),'firmware/src/felucca.c','-o',dest],f'asm-{name}-{owned_mode}',cwd=tree);outputs.append(re.sub(r'^# [0-9]+ .*\n','',dest.read_text(),flags=re.M))
 assert outputs[0]==outputs[1],owned_mode
res['default_off_tu']='IDENTICAL ordinary, ALPHA, and ALPHA+T2+T3 profiles'

for name,tree,flags in [('parent',b,['-DFELUCCA_GRAINSTORM_MORPH=1','-DFELUCCA_GRAINSTORM_MEMORY=1','-DFELUCCA_GRAINSTORM_CONDUCTING=1','-DFELUCCA_GRAINSTORM_SPACE=1','-DFELUCCA_GRAINSTORM_CHAOS=1','-DFELUCCA_GRAINSTORM_MOTION=1','-DFELUCCA_GRAINSTORM_CONDUCTOR=1','-DFELUCCA_GRAINSTORM_COUNTERPOINT=1','-DFELUCCA_GRAINSTORM_RELEASE=1','-DFELUCCA_GRAINSTORM_HOLD=1','-DFELUCCA_GRAINSTORM_ALPHA=1',*owned]),('hold',r,on)]:
 s=(tree/'tests/grainstorm_alpha_test.c').read_text();s=s[:s.index('int main(void)')].replace('"ownership_shadow_test.c"','"'+str(tree/'tests/ownership_shadow_test.c')+'"');(o/'grainstorm_alpha_test_no_main.h').write_text(s)
 run(['cc','-Os','-w','-Wno-implicit-function-declaration','-ffp-contract=off','-I'+str(o),'-Ibuild/gen','-Ifirmware/src','-Itests',*flags,'-fstack-usage','tests/grainstorm_a2_test.c','-lm','-o',o/('native-'+name)],'native-build-'+name,cwd=tree)
 res['sections_'+name]=run(['size','-A',o/('native-'+name)],'sections-'+name)
 res['symbols_'+name]=run(['nm','-S','--size-sort',o/('native-'+name)],'symbols-'+name)
res['stack']={p.name:p.read_text() for p in o.glob('*.su')}
(o/'results.json').write_text(json.dumps(res,indent=2)+'\n');print('96 exact-parent PCM/state pairs; ordinary and ALPHA default-off TU identity PASS')
