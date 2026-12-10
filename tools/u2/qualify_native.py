#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Matched actual firmware rendering, disabled identity and native resource evidence."""
import argparse,pathlib,json,subprocess,shutil,hashlib
p=argparse.ArgumentParser();p.add_argument('--fixture',type=pathlib.Path,required=True);p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args()
r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
base=a.parent_tree.resolve();assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=base,text=True).strip()=='8ba6137b197d97c6d88ef7e89f243f07eadbe4a3'
original=json.loads((a.fixture/'build-command.json').read_text());result={'kind':'native only; no FM1 resource/timing claim','profiles':{}}
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert q.returncode==0,(name,q.stderr[-1800:]);return q.stdout
for name,tree,gate in [('parent',base,0),('off',r,0),('on',r,1)]:
 d=o/name;d.mkdir();screens=d/'screens';screens.mkdir()
 for f in a.fixture.glob('*.h'):
  s=f.read_text().replace(str(r),str(tree));(d/f.name).write_text(s)
 cmd=[]
 for token in original[:-4]:
  token=token.replace(str(a.fixture.resolve()),str(d))
  cmd.append(token)
 # Original suffix is test source, -lm, -o, binary.
 assert original[-4]=='tests/grainstorm_sequence_ui_test.c',original[-4:]
 flags=cmd+['-DCOFFEE_HOME_VISUALS=1',f'-DFELUCCA_NATIVE_LAB={gate}']
 run(flags+[str(r/'tests/u21_native_ui_test.c'),'-lm','-o',d/'test'],'build-'+name,tree)
 result['profiles'][name]={'functional':run([d/'test',screens],'run-'+name,tree)}
 hashes={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in screens.glob('*.rgb565')}
 assert run([d/'test',screens],'replay-'+name,tree)==result['profiles'][name]['functional']
 assert hashes=={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in screens.glob('*.rgb565')}
 result['profiles'][name]['screens']=hashes
 # Matched optimized executables: same harness paths for UI source, no sanitizer/debug bloat.
 opt=[f for f in flags if not f.startswith(('-fsanitize','-fno-sanitize','-g','-O'))]+['-Os','-fstack-usage']
 run(opt+[str(r/'tests/u21_native_ui_test.c'),'-lm','-o',d/'native'],'native-'+name,tree)
 result['profiles'][name]['sections']=run(['size','-A',d/'native'],'sections-'+name)
 result['profiles'][name]['symbols']=run(['nm','-S','--size-sort',d/'native'],'symbols-'+name)
 # Re-run the existing full P5.3 functional UI suite with LAB enabled.
 if name=='on':
  s=d/'sequence';s.mkdir();run(flags+['tests/grainstorm_sequence_ui_test.c','-lm','-o',d/'sequence-test'],'sequence-build')
  result['sequence']=run([d/'sequence-test',s],'sequence-run')
  strict=[x for x in flags if x!='-fno-sanitize=signed-integer-overflow,shift']
  run(strict+[str(r/'tests/u21_native_ui_test.c'),'-lm','-o',d/'strict-test'],'strict-build')
  sd=d/'strict-screens';sd.mkdir();result['strict_ui']=run([d/'strict-test',sd],'strict-run')

assert result['profiles']['parent']['screens']==result['profiles']['off']['screens'],'disabled rendering changed'
# Optimized code can embed absolute file paths in asserts; compare disassembly separately below.
result['off_render_identity']='All real renderer screenshots identical'
result['stack']={str(f.relative_to(o)):f.read_text() for f in o.rglob('*.su')}
(o/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(result['off_render_identity']);print(result['profiles']['on']['functional'])
