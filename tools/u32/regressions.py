#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Focused existing UI/publication/ownership histories, with LAB enabled; no golden edits."""
import argparse,pathlib,json,subprocess,hashlib,ast,re
p=argparse.ArgumentParser();p.add_argument('--fixture',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);a=p.parse_args();r=pathlib.Path(__file__).resolve().parents[2];o=a.out.resolve();assert not o.exists();o.mkdir(parents=True);result={}
def run(c,n):
 c=list(map(str,c));q=subprocess.run(c,cwd=r,capture_output=True,text=True,timeout=900);(o/(n+'.log')).write_text(q.stdout+q.stderr);(o/(n+'-command.json')).write_text(json.dumps(c));assert not q.returncode,(n,q.stderr[-1800:]);return q.stdout
original=json.loads((a.fixture/'build-command.json').read_text());base=original[:-4]+['-DFELUCCA_NATIVE_LAB=1','-DCOFFEE_HOME_VISUALS=1','-DU22_CANDIDATE=1']
for src,name in [('tests/grainstorm_sequence_ui_test.c','sequence'),('tests/grainstorm_morph_ui_test.c','morph'),('tests/u22_native_ui_test.c','u22'),('tests/u31_fx_ui_test.c','u31')]:
 if not (r/src).exists() and name=='u22':src='tests/u22_personality_ui_test.c'
 d=o/name;d.mkdir();run(base+[src,'-lm','-o',d/'test'],name+'-build');shots=d/'screens';shots.mkdir();result[name]={'stdout':run([d/'test',shots],name),'screens':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in shots.glob('*.rgb565')}}
 assert run([d/'test',shots],name+'-replay')==result[name]['stdout']
 if name in ['u22','u31']:
  ref=r/('docs/qualification/u22/native-ui.json' if name=='u22' else 'docs/qualification/u31/renderer.json')
  expected=json.loads(ref.read_text())['profiles']['on']['screens'];assert result[name]['screens']==expected,(name,'changed preserved capture')
  result[name]['preserved_capture_count']=len(expected)
# Existing CPU2 history generator and tests, narrowed explicitly to 32 histories.
s=(r/'tests/run_grainstorm_sequence_cpu2.py').read_text();s=s[:s.index('for mode in range(4):')]
s=s.replace("r=pathlib.Path(__file__).resolve().parents[1]",'r=pathlib.Path('+repr(str(r))+')').replace("run(f+[o/'cpu2.c'", "f+=['-DFELUCCA_NATIVE_LAB=1']\nrun(f+[o/'cpu2.c'")
s+='''
for mode in range(4):
 for fault in range(4):
  for relation in [0,2]:
   name=f'{mode}-{fault}-rot-{relation}-1';v=run([o/'cpu2',str(fault),'rot',str(mode),str(relation),'1'],name);assert run([o/'cpu2',str(fault),'rot',str(mode),str(relation),'1'],name+'-replay')==v;res[name]=v
(o/'results.json').write_text(json.dumps({'cases':res,'scope':'32 existing CPU2/fallback/ownership histories, laboratory enabled'},indent=2)+'\\n')
'''
(o/'cpu2-runner.py').write_text(s);result['cpu2']=run(['python3',o/'cpu2-runner.py','--out',o/'cpu2'],'cpu2-runner')
(o/'results.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS: existing SEQUENCE/MORPH, U22/U31 capture preservation, 32 CPU2 histories + replay')
