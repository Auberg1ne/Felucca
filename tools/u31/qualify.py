#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,json,subprocess,hashlib,os
p=argparse.ArgumentParser();p.add_argument('--fixture',type=pathlib.Path,required=True);p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists();o.mkdir(parents=True);b=a.parent_tree.resolve();assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='fa7de2d5d4470fc9e88226fa1e25037617237687'
original=json.loads((a.fixture/'build-command.json').read_text());result={'scope':'native UI, not FM1','profiles':{}}
def run(cmd,name,tree=r,env=None,required=True):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,env=env,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));
 if required:assert q.returncode==0,(name,q.stderr[-1800:])
 return q
for name,tree,gate in [('parent',b,1),('off-parent',b,0),('off',r,0),('on',r,1)]:
 d=o/name;d.mkdir();shots=d/'screens';shots.mkdir()
 for f in a.fixture.glob('*.h'):(d/f.name).write_text(f.read_text().replace(str(r),str(tree)))
 flags=[x.replace(str(a.fixture.resolve()),str(d)) for x in original[:-4] if not x.startswith(('-fsanitize','-fno-sanitize','-g','-O'))]+['-Os','-fstack-usage','-DCOFFEE_HOME_VISUALS=1',f'-DFELUCCA_NATIVE_LAB={gate}']
 run(flags+[str(r/'tests/u31_fx_ui_test.c'),'-lm','-o',d/'native'],'native-'+name,tree)
 q=run([d/'native',shots],'run-'+name,tree);hashes={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in shots.glob('*.rgb565')};result['profiles'][name]={'functional':q.stdout,'screens':hashes,'noncoffee':hashlib.sha256((shots/'noncoffee.bin').read_bytes()).hexdigest(),'draw_counts':[x for x in q.stdout.splitlines() if x.startswith('DRAW ')]}
 assert run([d/'native',shots],'replay-'+name,tree).stdout==q.stdout
 strict=[x for x in flags if not x.startswith(('-O','-fstack'))]+['-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all']
 if name in ['parent','on']:
  run(strict+[str(r/'tests/u31_fx_ui_test.c'),'-lm','-o',d/'strict'],'strict-build-'+name,tree)
  sd=d/'strict-screens';sd.mkdir();q=run([d/'strict',sd],'strict-'+name,tree,{**os.environ,'U31_LAB_ONLY':'1'},required=False)
  result[name+'_strict']={'exit':q.returncode,'stdout':q.stdout,'stderr':q.stderr}
  if name=='on':assert q.returncode==0,q.stderr
assert result['profiles']['parent']['noncoffee']==result['profiles']['on']['noncoffee']
assert result['profiles']['off-parent']['screens']==result['profiles']['off']['screens']
assert result['profiles']['parent']['draw_counts']==result['profiles']['on']['draw_counts']
result['stack']={str(f.relative_to(o)):f.read_text() for f in o.rglob('*.su')}
(o/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(result['profiles']['on']['functional'].splitlines()[-1]);print('PASS default-off/non-COFFEE pixels and identical LCD counts; strict new LAB renderer; parent strict result retained')
