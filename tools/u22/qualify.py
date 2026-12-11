#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import argparse,pathlib,json,subprocess,hashlib
p=argparse.ArgumentParser();p.add_argument('--fixture',type=pathlib.Path,required=True);p.add_argument('--parent-tree',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists() and not o.is_relative_to(r);o.mkdir(parents=True)
b=a.parent_tree.resolve();assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=b,text=True).strip()=='ae7bd855266b0923029c4b10c7041e4d7d2fbd04'
original=json.loads((a.fixture/'build-command.json').read_text());result={'kind':'native renderer, not physical FM1','profiles':{}}
def run(cmd,name,tree=r):
 q=subprocess.run(list(map(str,cmd)),cwd=tree,capture_output=True,text=True,timeout=900);(o/(name+'.log')).write_text(q.stdout+q.stderr);(o/(name+'-command.json')).write_text(json.dumps(list(map(str,cmd))));assert q.returncode==0,(name,q.stderr[-1800:]);return q.stdout
for name,tree,gate in [('parent',b,1),('off-parent',b,0),('off',r,0),('on',r,1)]:
 d=o/name;d.mkdir();shots=d/'screens';shots.mkdir()
 for f in a.fixture.glob('*.h'):(d/f.name).write_text(f.read_text().replace(str(r),str(tree)))
 flags=[x.replace(str(a.fixture.resolve()),str(d)) for x in original[:-4]]+['-DCOFFEE_HOME_VISUALS=1',f'-DFELUCCA_NATIVE_LAB={gate}']
 if tree==r:flags+=['-DU22_CANDIDATE=1']
 # Strict ASan/UBSan for new idle/UI paths, without inherited whole-DSP exceptions.
 flags=[x for x in flags if x!='-fno-sanitize=signed-integer-overflow,shift']
 run(flags+[str(r/'tests/u22_native_ui_test.c'),'-lm','-o',d/'test'],'build-'+name,tree)
 stdout=run([d/'test',shots],'run-'+name,tree);result['profiles'][name]={'functional':stdout,'screens':{f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in shots.glob('*.rgb565')},'noncoffee':hashlib.sha256((shots/'noncoffee.bin').read_bytes()).hexdigest()}
 assert run([d/'test',shots],'replay-'+name,tree)==stdout
 assert result['profiles'][name]['screens']=={f.name:hashlib.sha256(f.read_bytes()).hexdigest() for f in shots.glob('*.rgb565')}
 opt=[x for x in flags if not x.startswith(('-fsanitize','-fno-sanitize','-g','-O','-DU22_CANDIDATE'))]+['-Os','-fstack-usage']
 run(opt+[str(r/'tests/u22_native_ui_test.c'),'-lm','-o',d/'native'],'native-'+name,tree)
 result['profiles'][name]['sections']=run(['size','-A',d/'native'],'sections-'+name)
 # Actual LCD transfer counters, excluding final profile-specific test check count.
 result['profiles'][name]['draw_counts']=[x for x in stdout.splitlines() if x.startswith('DRAW ')]
assert result['profiles']['parent']['noncoffee']==result['profiles']['on']['noncoffee'],'non-COFFEE changed'
assert result['profiles']['off-parent']['screens']==result['profiles']['off']['screens'],'default-off captures changed'
assert result['profiles']['parent']['draw_counts']==result['profiles']['on']['draw_counts'],'LCD transfers/pixels increased or changed'
result['stack']={str(f.relative_to(o)):f.read_text() for f in o.rglob('*.su')}
(o/'results.json').write_text(json.dumps(result,indent=2)+'\n');print(result['profiles']['on']['functional'].splitlines()[-1]);print('PASS: exact non-COFFEE pixels, default-off captures, identical LCD operation/pixel counts')
